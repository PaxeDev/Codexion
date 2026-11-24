/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:50 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/23 15:52:56 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */
#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdbool.h>
# include <stdlib.h>
# include <limits.h>
# include <string.h>
# include <stdio.h>
# include <sys/time.h>
# include <unistd.h>
# include <time.h>

typedef struct s_sim	t_sim;
typedef struct s_dongle	t_dongle;

/*It depicts a coder standing in line
	to request a specific dongle.*/
typedef struct s_heap_node
{
	size_t				coder_id;
	long				priority;
	long				arrival_seq;
	struct s_dongle		*paired_dongle;
}						t_heap_node;

/*Manages the set of records (t_heap_node) waiting for a dongle.*/
typedef struct s_heap
{
	t_heap_node	*nodes;
	size_t		size;
	size_t		capacity;
}				t_heap;

/*Model each physical USB dongle. There are as many as there are coders.*/
typedef struct s_dongle
{
	size_t			id;
	int				ready;
	bool			is_taken;
	long			available_at;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	t_heap			wait_queue;
}					t_dongle;

/* Represents a coder thread; links shared dongles and root simulation */
typedef struct s_coder
{
	size_t			id;
	int				ready;
	pthread_t		thread;
	t_dongle		*left_dongle;
	t_dongle		*right_dongle;
	long			last_compile_start;
	int				compile_count;
	pthread_mutex_t	state_mutex;
	t_sim			*sim;
}					t_coder;

typedef enum e_scheduler
{
	CDX_FIFO,
	CDX_EDF
}	t_scheduler;

typedef struct s_sim
{
	size_t			num_coders;
	int				mutexes_ready;
	long			time_to_burnout;
	long			time_to_compile;
	long			time_to_debug;
	long			time_to_refactor;
	int				must_compile;
	long			cooldown;
	long			start_time;
	long			next_seq;
	t_scheduler		scheduler;
	bool			is_stopped;
	pthread_mutex_t	seq_mutex;
	pthread_mutex_t	stop_mutex;
	pthread_mutex_t	log_mutex;
	t_dongle		*dongles;
	t_coder			*coders;
}					t_sim;

bool	parse_args(int argc, char **argv, t_sim *sim);
long	get_time_ms(void);
bool	is_sim_stopped(t_sim *sim);
void	set_sim_stopped(t_sim *sim);
void	precise_usleep(long duration_ms, t_sim *sim);
long	print_status(t_coder *coder, const char *status, bool is_burnout);
bool	heap_push(t_heap *heap, t_heap_node node);
bool	heap_remove_coder(t_heap *heap, size_t coder_id);
void	release_dongle(t_dongle *dongle, long cooldown);
bool	acquire_both_dongles(t_coder *coder, t_heap_node req);
void	*coder_routine(void *arg);
void	*monitor_routine(void *arg);
void	wake_all_dongles(t_sim *sim);
#endif
